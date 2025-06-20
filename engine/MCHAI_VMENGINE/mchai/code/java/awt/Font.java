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
*  Task/Module Name    :  java.awt.Font object implementation
*  File Name           :  Font.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   kings  $$Date:   Aug 06 2003 12:17:20  $
*
******************************************************************************/

package java.awt;

import java.io.*;
import java.awt.font.*;

/**
 * <p>
 * The Font class represents fonts, which are used to render text in a visible way.
 * </p>
 *
 * <h3>Interfaces not implemented</h3>
 *
 * <li><code>java.io.Serializable</code></li>
 *
 * <h3>SuperClasses not implemented</h3>
 *
 * <p>None </p>
 *
 * <h3>Local Methods not implemented</h3>
 *
 * <li><code>Font(Map attributes)</code></li>
 * <li><code>java.awt.peer.FontPeer getPeer()</code></li>
 * <li><code>Font getFont(Map attributes)</code></li>
 * <li><code>Font createFont(int fontFormat,InputStream fontStream)</code></li>
 * <li><code>AffineTransform getTransform()                       </code></li>
 * <li><code>String getFamily(Locale l)</code></li>
 * <li><code>String getFontName(Locale l)</code></li>
 * <li><code>float getSize2D()</code></li>
 * <li><code>Font getFont(String nm)</code></li>
 * <li><code>Font getFont(String nm,Font font)</code></li>
 * <li><code>int getNumGlyphs()</code></li>
 * <li><code>int getMissingGlyphCode()</code></li>
 * <li><code>Map getAttributes()</code></li>
 * <li><code>AttributedCharacterIterator.Attribute[] getAvailableAttributes()</code></li>
 * <li><code>Font deriveFont(int style,float size)</code></li>
 * <li><code>Font deriveFont(int style,AffineTransform trans)</code></li>
 * <li><code>Font deriveFont(float size) </code></li>
 * <li><code>Font deriveFont(AffineTransform trans)</code></li>
 * <li><code>Font deriveFont(Map attributes)</code></li>
 * <li><code>int canDisplayUpTo(CharacterIterator iter,int start,int limit)</code></li>
 * <li><code>float getItalicAngle()</code></li>
 * <li><code>LineMetrics getLineMetrics(CharacterIterator ci,int beginIndex,int limit,FontRenderContext frc)</code></li>
 * <li><code>Rectangle2D getMaxCharBounds(FontRenderContext frc)</code></li>
 * <li><code>GlyphVector createGlyphVector(FontRenderContext frc,String str)</code></li>
 * <li><code>GlyphVector createGlyphVector(FontRenderContext frc,char[] chars)</code></li>
 * <li><code>GlyphVector createGlyphVector(FontRenderContext frc,CharacterIterator ci)</code></li>
 * <li><code>GlyphVector createGlyphVector(FontRenderContext frc,int[] glyphCodes)</code></li>
 * <li><code>GlyphVector layoutGlyphVector(FontRenderContext frc,char[] text,int start,int limit,int flags)</code></li>
 *
 * <h3>NDS Specific Methods Added</h3>
 *
 * <li><code>Font deriveFont( int style, int size )</code></li>
 *
 */

public
class Font
{
	/**
	 * The underlying native font implementation.
	 */
	private
	com.nds.core.awt.NativeFontWrapper	nativeFont;

    /**
     * The plain style constant.
     */
    public static final int PLAIN	= 0;

    /**
     * The bold style constant.  This can be combined with the other style
     * constants (except PLAIN) for mixed styles.
     */
    public static final int BOLD	= 1;

    /**
     * The italicized style constant.  This can be combined with the other
     * style constants (except PLAIN) for mixed styles.
     */
    public static final int ITALIC	= 2;

    /**
     * The baseline used in most Roman scripts when laying out text
     */
    public static final int ROMAN_BASELINE = 0;

    /**
     * The baseline used in ideographic scripts like Chinese, Japanese,
     * and Korean when laying out text
     */
    public static final int CENTER_BASELINE = 1;

    /**
     * The baseline used in Devanagiri and similar scripts when laying
     * out text
     */
    public static final int HANGING_BASELINE = 2;

    /**
     * Create a Font of type TRUETYPE.
     * In future other types may be added to support other font types.
     */

    public static final int TRUETYPE_FONT = 0;

	/* ******************************************************************** */

    /**
     * The logical name of this <code>Font</code>, as passed to the
     * constructor.
     *
     * @see #getName
     */
    protected String name;

    /**
     * The style of this <code>Font</code>, as passed to the constructor.
     * This style can be PLAIN, BOLD, ITALIC, or BOLD+ITALIC.
     * @see #getStyle()
     */
    protected int style;

    /**
     * The point size of this <code>Font</code>, rounded to integer.
     * @see #getSize()
     */
    protected int size;

	/* ******************************************************************** */

	private
	void initialiseFont()
	{
		nativeFont = new com.nds.core.awt.NativeFontWrapper( name, size, this );
//[FEATURE_NOT_SUPPORTED_FOR_FUSION_ITV_START]//
		if (( style & BOLD ) != 0 ) nativeFont.setBold();
		if (( style & ITALIC ) != 0 ) nativeFont.setItalic();
//[FEATURE_NOT_SUPPORTED_FOR_FUSION_ITV_END]//
	}

	/* ******************************************************************** */

    /**
     * Creates a new <code>Font</code> from the specified name, style and
     * point size.
	 *
     * @param name the font name.  This can be a logical font name or a
     * font face name.
	 *
     * @param style the style constant for the <code>Font</code>
     * The style argument is an integer bitmask that may
     * be PLAIN, or a bitwise union of BOLD and/or ITALIC
     * (for example, ITALIC or BOLD|ITALIC). Any other
     * bits set in the style parameter are ignored.
     * If the style argument does not conform to one of the expected
     * integer bitmasks then the style is set to PLAIN.
	 *
     * @param size the point size of the <code>Font</code>
     */
	public
	Font( String name, int style, int size )
	{
		this.name	=	name;
		this.style	=	style;
		this.size	=	size;
		initialiseFont();
	}

    /**
     * Returns the family name of this <code>Font</code>.  For example,
     * Helvetica could be returned as a family name for the font
     * face name of Helvetica Bold.
     * Use <code>getName</code> to get the logical name of the font.
     * Use <code>getFontName</code> to get the font face name of the font.
     * @return a <code>String</code> that is the family name of this
     *		<code>Font</code>.
     * @see #getName
     * @see #getFontName
     */
	public
	String getFamily()
	{
		return "#fontFamily";
	}

    /**
     * Returns the postscript name of this <code>Font</code>.
     * Use <code>getFamily</code> to get the family name of the font.
     * Use <code>getFontName</code> to get the font face name of the font.
     * @return a <code>String</code> representing the postscript name of
     *		this <code>Font</code>.
     */
	public
	String getPSName()
	{
		return "#psName";
	}

    /**
     * Returns the logical name of this <code>Font</code>.
     * Use <code>getFamily</code> to get the family name of the font.
     * Use <code>getFontName</code> to get the font face name of the font.
     * @return a <code>String</code> representing the logical name of
     *		this <code>Font</code>.
     * @see #getFamily
     * @see #getFontName
     */
	public
	String getName()
	{
		return name;
	}

    /**
     * Returns the font face name of this <code>Font</code>.  For example,
     * Helvetica Bold could be returned as a font face name.
     * Use <code>getFamily</code> to get the family name of the font.
     * Use <code>getName</code> to get the logical name of the font.
     * @return a <code>String</code> representing the font face name of
     *		this <code>Font</code>.
     * @see #getFamily
     * @see #getName
     */
	public
	String getFontName()
	{
		return name;
	}

    /**
     * Returns the style of this <code>Font</code>.  The style can be
     * PLAIN, BOLD, ITALIC, or BOLD+ITALIC.
     * @return the style of this <code>Font</code>
     * @see #isPlain
     * @see #isBold
     * @see #isItalic
     */
	public
	int getStyle()
	{
		return style;
	}

    /**
     * Returns the point size of this <code>Font</code>, rounded to
     * an integer.
     * Most users are familiar with the idea of using <i>point size</i> to
     * specify the size of glyphs in a font. This point size defines a
     * measurement between the baseline of one line to the baseline of the
     * following line in a single spaced text document. The point size is
     * based on <i>typographic points</i>, approximately 1/72 of an inch.
     * <p>
     * The Java(tm)2D API adopts the convention that one point is
     * equivalent to one unit in user coordinates.  When using a
     * normalized transform for converting user space coordinates to
     * device space coordinates 72 user
     * space units equal 1 inch in device space.  In this case one point
     * is 1/72 of an inch.
     * @return the point size of this <code>Font</code> in 1/72 of an
     *		inch units.
	 */
	public
	int getSize()
	{
		return nativeFont.getHeight();
	}

    /**
     * Indicates whether or not this <code>Font</code> object's style is
     * PLAIN.
     * @return    <code>true</code> if this <code>Font</code> has a
     * 		  PLAIN sytle;
     *            <code>false</code> otherwise.
     * @see       java.awt.Font#getStyle
     */
    public
	boolean isPlain()
	{
		return style == 0;
    }

    /**
     * Indicates whether or not this <code>Font</code> object's style is
     * BOLD.
     * @return    <code>true</code> if this <code>Font</code> object's
     *		  style is BOLD;
     *            <code>false</code> otherwise.
     * @see       java.awt.Font#getStyle
     */
    public
	boolean isBold()
	{
		return (style & BOLD) != 0;
    }

    /**
     * Indicates whether or not this <code>Font</code> object's style is
     * ITALIC.
     * @return    <code>true</code> if this <code>Font</code> object's
     *		  style is ITALIC;
     *            <code>false</code> otherwise.
     * @see       java.awt.Font#getStyle
     */
    public
	boolean isItalic()
	{
		return (style & ITALIC) != 0;
    }

    /**
     * Returns false. NDS Does not currently support font transforms.
     */
	public
	boolean isTransformed()
	{
		return false;
	}

    /**
     * Returns the <code>Font</code> that the <code>str</code>
     * argument describes.  If <code>str</code> is <code>null</code>,
     * a new <code>Font</code> is returned with the name "default", a
     * size of 12 and a PLAIN style.
     * @param str the name of the font, or <code>null</code>
     * @return the <code>Font</code> object that <code>str</code>
     *		describes, or a new default <code>Font</code> if
     *          <code>str</code> is <code>null</code>.
     */
    public static Font decode(String str)
	{
		String fontName = str;
		String fontSizeStr;
		int index;
		int fontSize = 12;
		int fontStyle = Font.PLAIN;

        if (str == null)
		{
            return new Font("dialog", fontStyle, fontSize);
        }

		int i = str.indexOf('-');
		if (i >= 0)
		{
 		    fontName = str.substring(0, i);
			str = str.substring(i+1);
			str = str.toLowerCase(); // name may be in upper/lower causing incorrect style matching

			index = str.indexOf ( "bold-italic" );

			if ( index != -1 )
			{
				fontStyle = Font.BOLD | Font.ITALIC;
			}

			if ( index == -1 )
			{
				index = str.indexOf ( "bolditalic" );
				if (index != -1)
				{
					fontStyle = Font.BOLD | Font.ITALIC;
				}
			}

			if ( index == -1 )
			{
				index = str.indexOf ( "bold" );
				if ( index != -1 )
				{
					fontStyle = Font.BOLD;
				}
			}

			if ( index == -1 )
			{
				index = str.indexOf ( "italic" );
				if (index != -1)
				{
					fontStyle = Font.ITALIC;
				}
			}

			index = str.lastIndexOf ( '-' );

			if ( index != -1 )
			{
				str = str.substring(index+1);
			}

			try
			{
				fontSize = Integer.valueOf(str).intValue();
			} catch (NumberFormatException e) {
			}

		} else if ( i == -1 )
		{
			fontStyle = Font.PLAIN;
			fontSize = 12;

			str = str.toLowerCase();
			index = str.indexOf ( "bolditalic" );
			if (index != -1 )
			{
				fontStyle = Font.BOLD | Font.ITALIC;
			}

			if ( index == -1 )
			{
				index = str.indexOf ( "bold italic" );
				if ( index != -1 )
				{
					fontStyle = Font.BOLD | Font.ITALIC;
				}
			}

			if ( index == -1 )
			{
				index = str.indexOf ("bold");

				if ( index != -1 )
				{
					fontStyle = Font.BOLD;
				}
			}

			if ( index == -1 )
			{
				index = str.indexOf  ("italic");
				if ( index != -1 ) fontStyle = Font.ITALIC;
			}

			if ( index != -1 )
			{  // found a style
				fontName = fontName.substring(0, index );
				fontName = fontName.trim();
			}

			index = str.lastIndexOf ( ' ' );

			if ( index != -1 )
			{
				fontSizeStr = str.substring ( index );
				fontSizeStr = fontSizeStr.trim();
				try
				{
					fontSize = Integer.valueOf(fontSizeStr).intValue();
				} catch (NumberFormatException e) {
				}
			}
		}
		return new Font(fontName, fontStyle, fontSize);
    }

    /**
     * Returns a hashcode for this <code>Font</code>.
     * @return     a hashcode value for this <code>Font</code>.
     */
    public int hashCode()
	{
		return name.hashCode() ^ style ^ size;
    }

    /**
     * Compares this <code>Font</code> object to the specified
     * <code>Object</code>.
     * @param obj the <code>Object</code> to compare.
     * @return <code>true</code> if the objects are the same;
     *		<code>false</code> otherwise.
     */
	public
	boolean equals( Object obj )
	{
		boolean rc = false;
		if ( obj != null )
		{
			if ( obj instanceof Font )
			{
				Font f = (Font)obj;
				if ( ( size == f.size ) && ( style == f.style ) && ( f.hashCode() == hashCode() ) )
				{
					rc = true;
				}
			}
		}
		return rc;
	}

    /**
     * Converts this <code>Font</code> object to a <code>String</code>
     * representation.
     * @return     a <code>String</code> representation of this
     *		<code>Font</code> object.
     */
    public
	String toString()
	{
		String	strStyle;

		if (isBold())
		{
		    strStyle = isItalic() ? "bolditalic" : "bold";
		} else {
			strStyle = isItalic() ? "italic" : "plain";
		}
		return getName() + "[family=" + getFamily() + ",name=" + name + ",style=" + strStyle + ",size=" + size + "]";
    }

    /**
     * Returns the baseline appropriate for displaying this character.
     * <p>
     * Large fonts can support different writing systems, and each system can
     * use a different baseline.
     * The character argument determines the writing system to use. Clients
     * should not assume all characters use the same baseline.
     *
     * @param c a character used to identify the writing system
     * @return the baseline appropriate for the specified character.
     * @see #ROMAN_BASELINE
     * @see #CENTER_BASELINE
     * @see #HANGING_BASELINE
     */
	public
	byte getBaseLineFor( char c )
	{
		char[] s = new char[2];
		s[0] = c;
		s[1] = '\0';
		return (byte)nativeFont.getLineMetrics( new String( s ) ).getBaseLineIndex();
	}

    /**
     * Creates a new <code>Font</code> object by replicating the current
     * <code>Font</code> object and applying a new style to it.
     * @param style the style for the new <code>Font</code>
     * @return a new <code>Font</code> object.
     */
	public
	Font deriveFont( int style )
	{
		return new Font( this.name, style, this.size );
	}

    /**
     * Creates a new <code>Font</code> object by replicating this
     * <code>Font</code> object and applying a new style and size.
     * @param style the style for the new <code>Font</code>
     * @param size the size for the new <code>Font</code>
     * @return a new <code>Font</code> object.
     * <H3>This is NDS specific and not part of AWT</H3>
     */
	public
	Font deriveFont( int style, int size )
	{
		return new Font( this.name, style, size );
	}

    /**
     * Checks if this <code>Font</code> has a glyph for the specified
     * character.
     * @param c a unicode character code
     * @return <code>true</code> if this <code>Font</code> can display the
     *		character; <code>false</code> otherwise.
     */
	public
	boolean canDisplay( char c )
	{
		return true;
	}

    /**
     * Indicates whether or not this <code>Font</code> can display a
     * specified <code>String</code>.  For strings with Unicode encoding,
     * it is important to know if a particular font can display the
     * string. This method returns an offset into the <code>String</code>
     * <code>str</code> which is the first character this
     * <code>Font</code> cannot display without using the missing glyph
     * code. If the <code>Font</code> can display all characters, -1 is
     * returned.
     * @param str a <code>String</code> object
     * @return an offset into <code>str</code> that points
     *		to the first character in <code>str</code> that this
     *		<code>Font</code> cannot display; or <code>-1</code> if
     *		this <code>Font</code> can display all characters in
     *		<code>str</code>.
     */
	public
	int canDisplayUpTo( String str )
	{
		return -1;
	}

    /**
     * Indicates whether or not this <code>Font</code> can display
     * the characters in the specified <code>text</code>
     * starting at <code>start</code> and ending at
     * <code>limit</code>.  This method is a convenience overload.
     * @param text the specified array of characters
     * @param start the specified starting offset into the specified array
     *		of characters
     * @param limit the specified ending offset into the specified
     *		array of characters
     */
    public
	int canDisplayUpTo(char[] text, int start, int limit)
	{
		while (start < limit && canDisplay(text[start]))
		{
			++start;
		}
		return start;
    }

    /**
     * Checks whether or not this <code>Font</code> has uniform
     * line metrics.  A logical <code>Font</code> might be a
     * composite font, which means that it is composed of different
     * physical fonts to cover different code ranges.  Each of these
     * fonts might have different <code>LineMetrics</code>.  If the
     * logical <code>Font</code> is a single
     * font then the metrics would be uniform.
     * @return <code>true</code> if this <code>Font</code> has
     * uniform line metrics; <code>false</code> otherwise.
     */
	 public
	boolean hasUniformLineMetrics()
	{
		return true;
	}

    /**
     * Returns a {@link LineMetrics} object created with the specified
     * <code>String</code> and {@link FontRenderContext}.
     * @param str the specified <code>String</code>
     * @param frc the specified <code>FontRenderContext</code>
     * @return a <code>LineMetrics</code> object created with the
     * specified <code>String</code> and {@link FontRenderContext}.
     */
	public
	LineMetrics getLineMetrics( String str, FontRenderContext frc )
	{
		return nativeFont.getLineMetrics( str );
	}

    /**
     * Returns a <code>LineMetrics</code> object created with the
     * specified arguments.
     * @param str the specified <code>String</code>
     * @param beginIndex the initial offset of <code>str</code>
     * @param limit the end offset of <code>str</code>
     * @param frc the specified <code>FontRenderContext</code>
     * @return a <code>LineMetrics</code> object created with the
     * specified arguments.
     */
	public
	LineMetrics getLineMetrics( String str, int beginIndex, int limit, FontRenderContext frc )
	{
		return getLineMetrics( str.substring( beginIndex, limit ), frc );
	}

    /**
     * Returns a <code>LineMetrics</code> object created with the
     * specified arguments.
     * @param data a character array specifying the text
     * @param beginIndex the initial offset of <code>chars</code>
     * @param limit the end offset of <code>chars</code>
     * @param frc the specified <code>FontRenderContext</code>
     * @return a <code>LineMetrics</code> object created with the
     * specified arguments.
     */
	public
	LineMetrics getLineMetrics( char[] data, int beginIndex, int limit, FontRenderContext frc )
	{
		return getLineMetrics( new String( data, beginIndex, limit ), frc );
	}

    /**
     * Disposes the native <code>Font</code> object.
     */
	protected
	void finalize() throws Throwable
	{
		nativeFont.dispose();
	}

	/* ******************************************************************** */
}


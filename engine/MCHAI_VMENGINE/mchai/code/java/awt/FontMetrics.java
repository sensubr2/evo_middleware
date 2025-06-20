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
*  Task/Module Name    :  java.awt.FontMetrics object implementation
*  File Name           :  FontMetrics.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   kings  $$Date:   May 07 2003 16:46:50  $
*
******************************************************************************/

package java.awt;
import java.awt.font.*;

/**
 * <p>
 * The FontMetrics class defines a font metrics object, which encapsulates information about the rendering of a particular font on a particular screen. 
 * </p>
 *
 * <h3>Interfaces not implemented</h3>
 *
 * <li><code>java.io.Serializable</code></li>
 *
 * <h3>SuperClasses not implemented</h3>
 *
 * <p>None</p>
 *
 * <h3>Local Methods not implemented</h3>
 *
 * <li><code>LineMetrics getLineMetrics(CharacterIterator ci,int beginIndex,int limit,Graphics context)</code></li>
 * <li><code>Rectangle2D getMaxCharBounds(Graphics context)</code></li>
 *
 * <h3>NDS Specific Methods Added</h3>
 *
 * <p>None</p>
 *
 */

public abstract
class FontMetrics
{

    /**
     * The actual {@link Font} from which the font metrics are
     * created. 
     * This cannot be null.
     *
     * @see #getFont()
     */
    protected Font font;

    /**
     * Creates a new <code>FontMetrics</code> object for finding out
     * height and width information about the specified <code>Font</code> 
     * and specific character glyphs in that <code>Font</code>.
     * @param     font the <code>Font</code>
     */
    protected 
	FontMetrics( Font font ) 
	{
		this.font = font;
    }

    /**
     * Gets the <code>Font</code> described by this
     * <code>FontMetrics</code> object.
     * @return    the <code>Font</code> described by this 
     * <code>FontMetrics</code> object.
     */
    public 
	Font getFont() 
	{
		return font;
    }

    /**
     * Determines the <em>standard leading</em> of the 
     * <code>Font</code> described by this <code>FontMetrics</code>
     * object.  The standard leading, or
     * interline spacing, is the logical amount of space to be reserved
     * between the descent of one line of text and the ascent of the next
     * line. The height metric is calculated to include this extra space.
     * @return    the standard leading of the <code>Font</code>.
     * @see   #getHeight()
     * @see   #getAscent()
     * @see   #getDescent()
     */
    public 
	int getLeading() 
	{
		return 0;
    }

    /**
     * Determines the <em>font ascent</em> of the <code>Font</code> 
     * described by this <code>FontMetrics</code> object. The font ascent
     * is the distance from the font's baseline to the top of most
     * alphanumeric characters. Some characters in the <code>Font</code> 
     * might extend above the font ascent line.
     * @return     the font ascent of the <code>Font</code>.
     * @see        #getMaxAscent()
     */
    public 
	int getAscent() 
	{
		return font.getSize();
    }

    /**
     * Determines the <em>font descent</em> of the <code>Font</code> 
     * described by this
     * <code>FontMetrics</code> object. The font descent is the distance
     * from the font's baseline to the bottom of most alphanumeric
     * characters with descenders. Some characters in the
     * <code>Font</code> might extend
     * below the font descent line.
     * @return     the font descent of the <code>Font</code>.
     * @see        #getMaxDescent()
     */
    public 
	int getDescent() 
	{
		return 0;
    }

    /**
     * Gets the standard height of a line of text in this font.  This
     * is the distance between the baseline of adjacent lines of text.
     * It is the sum of the leading + ascent + descent.  There is no
     * guarantee that lines of text spaced at this distance are
     * disjoint; such lines may overlap if some characters overshoot
     * either the standard ascent or the standard descent metric.
     * @return    the standard height of the font.
     * @see       #getLeading()
     * @see       #getAscent()
     * @see       #getDescent()
     */
    public 
	int getHeight() 
	{
		return getLeading() + getAscent() + getDescent();
    }

    /**
     * Determines the maximum ascent of the <code>Font</code> 
     * described by this <code>FontMetrics</code> object.  No character 
     * extends further above the font's baseline than this height.
     * @return    the maximum ascent of any character in the 
     * <code>Font</code>.
     * @see       #getAscent()
     */
    public 
	int getMaxAscent() 
	{
		return getAscent();
    }

    /**
     * Determines the maximum descent of the <code>Font</code> 
     * described by this <code>FontMetrics</code> object.  No character 
     * extends further below the font's baseline than this height.
     * @return    the maximum descent of any character in the
     * <code>Font</code>.
     * @see       #getDescent()
     */
    public 
	int getMaxDescent() 
	{
		return getDescent();
    }

    /**
     * For backward compatibility only.
     * @see #getMaxDescent()
     * @deprecated As of JDK version 1.1.1,
     * replaced by <code>getMaxDescent()</code>.
     */
    public 
	int getMaxDecent() 
	{
		return getMaxDescent();
    }

    /**
     * Gets the maximum advance width of any character in this 
     * <code>Font</code>.  The advance is the
     * distance from the leftmost point to the rightmost point on the
     * string's baseline.  The advance of a <code>String</code> is    
     * not necessarily the sum of the advances of its characters.
     * @return    the maximum advance width of any character
     *            in the <code>Font</code>, or <code>-1</code> if the
     *            maximum advance width is not known.
     */
    public 
	int getMaxAdvance() 
	{
		return -1;
    }

    /**
     * Returns the advance width of the specified character in this 
     * <code>Font</code>.  The advance is the
     * distance from the leftmost point to the rightmost point on the
     * character's baseline.  Note that the advance of a
     * <code>String</code> is not necessarily the sum of the advances 
     * of its characters.
     * @param ch the character to be measured
     * @return    the advance width of the specified <code>char</code>
     *                 in the <code>Font</code> described by this
     *			<code>FontMetrics</code> object.
     * @see       #charsWidth(char[], int, int)
     * @see       #stringWidth(String)
     */
    public 
	int charWidth(int ch) 
	{
		return charWidth((char)ch);
    }

    /**
     * Returns the advance width of the specified character in this 
     * <code>Font</code>.  The advance is the
     * distance from the leftmost point to the rightmost point on the
     * character's baseline.  Note that the advance of a
     * <code>String</code> is not necessarily the sum of the advances 
     * of its characters.
     * @return     the advance width of the specified <code>char</code>
     *                  in the <code>Font</code> described by this 
     *			<code>FontMetrics</code> object.
     * @see        #charsWidth(char[], int, int)
     * @see        #stringWidth(String)
     */
    public 
	int charWidth(char ch) 
	{
		if (ch < 256) 
		{
			return getWidths()[ch];
		}
	
		char data[] = {ch};
		return charsWidth(data, 0, 1);
    }

    /**
     * Returns the total advance width for showing the specified 
     * <code>String</code> in this <code>Font</code>.  The advance
     * is the distance from the leftmost point to the rightmost point
     * on the string's baseline.  
     * <p>
     * Note that the total advance width returned from this method
     * does not take into account the rendering context.  Therefore, 
     * the anti-aliasing and fractional metrics hints can affect the
     * value of the advance,
     * instead of this method.  The advance of a <code>String</code> is
     * not necessarily the sum of the advances of its characters.
     * <p>
     * @param str the <code>String</code> to be measured
     * @return    the advance width of the specified <code>String</code>
     *                  in the <code>Font</code> described by this
     *			<code>FontMetrics</code>.
     * @see       #bytesWidth(byte[], int, int)
     * @see       #charsWidth(char[], int, int)
     */
    public 
	int stringWidth(String str) 
	{
		int len = str.length();
		char data[] = new char[len];
		str.getChars(0, len, data, 0);
		return charsWidth(data, 0, len);
    }

    /**
     * Returns the total advance width for showing the specified array
     * of characters in this <code>Font</code>.  The advance is the
     * distance from the leftmost point to the rightmost point on the
     * string's baseline.  The advance of a <code>String</code>
     * is not necessarily the sum of the advances of its characters.
     * This is equivalent to measuring a <code>String</code> of the
     * characters in the specified range.
     * @param data the array of characters to be measured
     * @param off the start offset of the characters in the array
     * @param len the number of characters to be measured from the array
     * @return    the advance width of the subarray of the specified
     *               <code>char</code> array in the font described by
     *               this <code>FontMetrics</code> object.
     * @see       #charWidth(int)
     * @see       #charWidth(char)
     * @see       #bytesWidth(byte[], int, int)
     * @see       #stringWidth(String)
     */
    public 
	int charsWidth(char data[], int off, int len) 
	{
		return stringWidth(new String(data, off, len));
    }

    /**
     * Returns the total advance width for showing the specified array
     * of bytes in this <code>Font</code>.  The advance is the
     * distance from the leftmost point to the rightmost point on the
     * string's baseline.  The advance of a <code>String</code>
     * is not necessarily the sum of the advances of its characters.  
     * This is equivalent to measuring a <code>String</code> of the
     * characters in the specified range.
     * @param data the array of bytes to be measured
     * @param off the start offset of the bytes in the array
     * @param len the number of bytes to be measured from the array
     * @return    the advance width of the subarray of the specified
     *               <code>byte</code> array in the <code>Font</code> 
     *			described by
     *               this <code>FontMetrics</code> object.
     * @see       #charsWidth(char[], int, int)
     * @see       #stringWidth(String)
     */
    public 
	int bytesWidth(byte data[], int off, int len) 
	{
		return stringWidth(new String(data, off, len));
    }

    /**
     * Gets the advance widths of the first 256 characters in the 
     * <code>Font</code>.  The advance is the
     * distance from the leftmost point to the rightmost point on the
     * character's baseline.  Note that the advance of a
     * <code>String</code> is not necessarily the sum of the advances 
     * of its characters.
     * @return    an array storing the advance widths of the
     *                 characters in the <code>Font</code>
     *                 described by this <code>FontMetrics</code> object.
     */
    public 
	int[] getWidths() 
	{
		int widths[] = new int[256];
		for (char ch = 0 ; ch < 256 ; ch++) 
		{
		    widths[ch] = charWidth(ch);
		}
		return widths;
    }

    /**
     * Checks to see if the <code>Font</code> has uniform line metrics.  A 
     * composite font may consist of several different fonts to cover
     * various character sets.  In such cases, the 
     * <code>FontLineMetrics</code> objects are not uniform.  
     * Different fonts may have a different ascent, descent, metrics and
     * so on.  This information is sometimes necessary for line 
     * measuring and line breaking.
     * @return <code>true</code> if the font has uniform line metrics;
     * <code>false</code> otherwise.
     * @see java.awt.Font#hasUniformLineMetrics()
     */
    public 
	boolean hasUniformLineMetrics() 
	{
        return font.hasUniformLineMetrics();
    }

    /**
     * Returns the {@link LineMetrics} object for the specified
     * <code>String</code> in the specified {@link Graphics} context.
     * @param str the specified <code>String</code>
     * @param context the specified <code>Graphics</code> context
     * @return a <code>LineMetrics</code> object created with the
     * specified <code>String</code> and <code>Graphics</code> context.
     * @see java.awt.Font#getLineMetrics(String, FontRenderContext)
     */
    public 
	LineMetrics getLineMetrics( String str, Graphics context) 
	{
        return font.getLineMetrics(str, null);
    }

    /**
     * Returns the {@link LineMetrics} object for the specified
     * <code>String</code> in the specified {@link Graphics} context.
     * @param str the specified <code>String</code>
     * @param beginIndex the initial offset of <code>str</code>
     * @param limit the length of <code>str</code>
     * @param context the specified <code>Graphics</code> context
     * @return a <code>LineMetrics</code> object created with the
     * specified <code>String</code> and <code>Graphics</code> context.
     * @see java.awt.Font#getLineMetrics(String, int, int, FontRenderContext)
     */
    public 
	LineMetrics getLineMetrics( String str,int beginIndex, int limit,Graphics context) 
	{
        return font.getLineMetrics(str, beginIndex, limit, null);
    }

    /**
     * Returns the {@link LineMetrics} object for the specified
     * character array in the specified {@link Graphics} context.
     * @param chars the specified character array
     * @param beginIndex the initial offset of <code>chars</code>
     * @param limit the length of <code>chars</code>
     * @param context the specified <code>Graphics</code> context
     * @return a <code>LineMetrics</code> object created with the
     * specified character array and <code>Graphics</code> context.
     * @see java.awt.Font#getLineMetrics(char[], int, int, FontRenderContext)
     */
    public 
	LineMetrics getLineMetrics(char [] chars,int beginIndex, int limit,Graphics context) 
	{
        return font.getLineMetrics(chars, beginIndex, limit, null);
    }

    /**
     * Returns a representation of this <code>FontMetrics</code>
     * object's values as a <code>String</code>.
     * @return    a <code>String</code> representation of this 
     * <code>FontMetrics</code> object.
     */
    public 
	String toString() 
	{
		return font.getName() + "[font=" + getFont() + "ascent=" + getAscent() + ", descent=" + getDescent() + ", height=" + getHeight() + "]";
    }

}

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
*  Task/Module Name    :  com.nds.core.daVinci.Font object implementation
*  File Name           :  Font.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14  $$Author:   mardella  $$Date:   Jun 03 2005 15:00:10  $
*
******************************************************************************/

package com.nds.core.daVinci;

/**
 * <p>Low level graphics : daVinci API (Fonts).</p>
 *
 * <p>This class describes a text styling and Font for use with daVinci.</p>
 *
 * <p>Fonts are mapped onto MHDK Core, the actual fonts available depend on the
 * deployment environment. (For instance, you are unlikely to get a simplified
 * Chinese font in a Spanish set-top-box.) As much as possible a suitable alternative
 * is provided for any font request - but there are limitations on what can be
 * achieved. Developers should be aware of their application target's abilities.
 * (Font should be available on the STB)</p>
 *
 * <h3>Notes on Font rendering</h3>
 * <p>DaVinci provides font metrics for ascent, descent etc. Rendering via a Davinci
 * canvas though, translates the X,Y parameters as top-left, not the start of the
 * baseline (like AWT). This provides a simpler interface. Note though, that text height
 * in pixels is calculated in the same manner for multiline display.</p>
 *
 * <p>There is no requirement for daVinci to be entirely accurate in font metric
 * measurements, what is required behaviour, is that no glyph shall ever have a pixel
 * height greater than getAscent() + getDescent(). The actual positioning of the baseline
 * is defined at a lower level, depending on font type etc.</p>
 *
 * <h3>Exceptions</h3>
 * <p>In addition to any exceptions marked within method descriptions - all
 * daVinci API calls are capable of throwing the following exceptions<p>
 *
 * <li>{@link java.lang.OutOfMemoryError}&nbsp;
 * Thrown if the daVinci engine cannot find enough memory to complete an operation.
 * </li>
 *
 * <li>{@link java.lang.IllegalArgumentException}&nbsp;
 * Thrown for a bad parameter, for instance a <code>null</code> reference when inappropriate,
 * a <code>negative</code> value which makes no sense (such as a pointSize).
 * </li>
 *
 * <li>{@link java.lang.Error}&nbsp;
 * Thrown by default when an error occurred which did not generate one of the above events.
 * </li>
 *
 */
public final
class Font
{
	/* ******************************************************************** */

	/**
	 * Scripts ID to bind the specified languages with Font. 
 	 * {@link com.nds.core.daVinci.Font#mapScripts(int scriptID[])}
	 *
	 */ 

	public static final int SCRIPT_ARABIC 	=  0;
	public static final int SCRIPT_BENGALI 	= 3;
	public static final int SCRIPT_DEFAULT 	= 14;
	public static final int SCRIPT_DEVANAGARI = 15;
	public static final int SCRIPT_GUJARATI 	=  20;
	public static final int SCRIPT_GURMUKHI 	=  21;
	public static final int SCRIPT_KANNADA 	=  27;
	public static final int SCRIPT_LATIN	 	=  31;
	public static final int SCRIPT_MALAYALAM =  33;
	public static final int SCRIPT_ORIYA	 	=  38;
	public static final int SCRIPT_TAMIL	 	=  50;
	public static final int SCRIPT_TELUGU  	=  51;
	public static final int SCRIPT_THAI	 	=  53;

		
	/**
	 * Native code's font reference.
	 */
	private
	int	nativeObjectReference		=	0;

	/**
	 * Execute the native code portion of a constructor for this object.
	 */
	private native void constructor( String name, int size );

	private native void natFontNativeFinalizer();
	/* ******************************************************************** */

    /* Package level constructor for creating a Font object given a font
       reference. A font reference is simply an integer representation
       of a native font structure pointer. */
    Font( int fontReference )
    {
        nativeObjectReference = fontReference;
    }

	/**
	 * Construct a new Font reference for the given font and point size. In the
	 * event of the <code>name</code> not being recognized, a best-guess match
	 * will be employed. If the named font is a non-scalable font, the closest
	 * possible pointsize match will be made.
	 *
	 * <p>A base font will have no stylings applied to it.</p>
	 *
	 * @param	name	name of font face to attempt a binding.
	 * @param	size	positive point size to attempt.
	 *
	 */
	public
	Font( String name, int size )
	{
        try
        {
		    constructor( name, size );
        }
        catch(OutOfMemoryError e)
        {
            /* CQ23518 WG : Font objects use CMM memory therefore if an out of memory
               exception occurs then force a garbage collect and try again */
            System.gc();
            constructor( name, size );
        }
	}

	/**
	 * Get the pixel width of a given character when using this font.
	 *
	 * @param	ch		Character to test.
	 * @return	Pixel width, or <code>-1</code> if the character could not be found.
	 */
	public native int charWidth( char ch );

	/**
	 * Get the pixel width of a given character string when using this font.
	 *
	 * @param	str		string to test.
	 *  String length should not be more than CUSTOM_MAX_STRING_BUFFER_SIZE.
	 *  Default value for CUSTOM_MAX_STRING_BUFFER_SIZE is 4K.
	 * @return	Pixel width; 0 if any error occurs.
	 * @throws IllegalArgumentException -
	 *             if String passed is more than configured length.
	 */
	public native int stringWidth( String str );

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * Modify this font styling to include <b>BOLD</b> if possible. If the underlying
	 * font cannot be rendered with this styling, no exception is raised, the request
	 * is simply ignored.The API is supported on specific platforms only.
	 */
	public native void setBold();

	/**
	 * Modify this font styling to include <i>ITALIC</i> if possible. If the underlying
	 * font cannot be rendered with this styling, no exception is raised, the request
	 * is simply ignored. The API is supported on specific platforms only.
	 */
	public native void setItalic();

	/**
	 * Modify this font styling to include <i>DROP SHADOW</i> if possible.
     * <p>This enables the font rendering engine Drop Shadow effect. This shadow is proportional
     * to the size of the font. Where a Drop Shadow effect is required this should be
     * used in preference the to {@link #setEdgeAlgorithm(int)} unless special formatting
     * is required for the specific font. The API is supported on specific platforms only.
     * </p>
	 */
	public native void setDropShadow();
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * Modify the point size of the registered font.
	 *
	 * @param	newSize		positive size requested. If the underlying font is non-scalable,
	 *						the closest available match will be used instead.
	 */
	public native void setSize( int newSize );

	/**
	 * Release native resources associated with this font object. Note that after calling
	 * a <code>dispose</code> method, the font object should no longer be used.
	 */
	public native void dispose();

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * Set font shadow edging. This is similar to {@link #setDropShadow()}.
     * <p>Used where a specific font requires extended edging characteristics. {@link #setDropShadow()}
     * may be used where the default font rendering engine Drop Shadow effect is required.
	 *
	 * @param	n		Edging algorithm selector.
	 *
	 * <p><ul><code>n == 0:</code> Use any special rendering properties specified by the Core Font. Such properties are hardcoded, and customer specific.</ul>
	 * <ul><code>n == 1:</code> Perform a drop shadow effect (using the canvas shadow color), of 1 pixel - regardless of point size.</ul>
	 * <ul><code>n >1  :</code> Perform a drop shadow effect (using the canvas shadow color), of 2 pixels - regardless of point size.</ul></p>
	 */
	public native void setEdgeAlgorithm( int n );
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * Get pixel leading for this font. Fonts whose glyphs use the entire area between ascent and
	 * descent, have a leading, which should be added to Y position when rendering multiline text.
	 * @return		pixel leading requirement for font.
	 */
	public native int getLeading();

	/**
	 * Get pixel ascent for this font. This is the Y measurement for pixels above the baseline when
	 * rendering.  Note that this is intended as a guideline, and is not guaranteed to be an
	 * accurate value; all that can be relied upon is that the total pixel height is no bigger than
	 * <code>getAscent() + getDescent()</code>.
	 *
	 * @return		pixel ascent.
	 */
	public native int getAscent();

	/**
	 * Get pixel descent for this font. This is the Y measurement for pixels below the baseline when
	 * rendering.  Note that this is intended as a guideline, and is not guaranteed to be an
	 * accurate value; all that can be relied upon is that the total pixel height is no bigger than
	 * <code>getAscent() + getDescent()</code>.
	 *
	 * @return		pixel descent.
	 */
	public native int getDescent();

	/**
	 * Get the actual point size of a font. Note that this value may be different than the size
	 * requested when building the font. Also note that pointsize may not be the same as pixel
	 * height of text. The total pixel height of a piece of text rendered in this font can be
	 * calculated as <code>getAscent() + getDescent()</code>, but note that this is an upper limit,
	 * to be used as a guideline; the real pixel height may be smaller.
	 *
	 * @return		actual font pointsize.
	 */
	public native int getSize();
	private native void natMapScripts(int[] scriptIds);
	/**
	 * Binds the specified scripts with Font. If no script is mapped, the default script which was set on font registration would be used.
	 * <p>On text rendering with multiple font set to a canvas, Font Engine would choose the appropriate font with respect to each character's script.</p>
	 * <li>A script is a collection of characters used to represent textual information in one or more languages.</li>
	 * <li>A single FONT can support one or more scripts</code></li>
	 * </p>
	 *
	 * <p>Note: This API has dependency on Font Engine, hence it may not be supported on all platforms. Please check project configuration for the support.
	 * If the support for auto selection of font is not available, then the API would consider the first font of the list.</p>
	 * @param   scriptID	   list of script's which would use this Font on text rendering.
	 * @see com.nds.core.daVinci.Font#SCRIPT_ARABIC
	 * @see com.nds.core.daVinci.Canvas#setFont(Font[] fonts)
	 */
	public void mapScripts(int[] scriptIds)
	{
		natMapScripts(scriptIds);
	}

	/* native api to return script ID for the given ISO language */
	private native int natGetScriptID(String isoLang);

	/**
	 * Returns the corresponding script ID for the given ISO language..
	 * <p>On text rendering with multiple font set to a canvas, Font Engine would choose the appropriate font with respect to each character's script.
	 * The scripts ID are {@link com.nds.core.daVinci.Font#mapScripts(int scriptID[])}.  </p>
	 * <p>Note: This API has dependency on Font Engine, hence it may not be supported on all platforms. Please check project configuration for the support.</p>
	 *
	 * @param	isoLang 	ISO language code.
	 * @return	Equivalent scriptID for the given isoLang. If equivalent scriptID is not found, will return SCRIPT_DEFAULT.
	 *
	 * @see com.nds.core.daVinci.Font#SCRIPT_ARABIC
	 * @see com.nds.core.daVinci.Font#mapScripts(int scriptID[])
	 */
	public int getScriptID(String isoLang)
	{
		return natGetScriptID(isoLang);
	}


	protected void finalize()
	{
		natFontNativeFinalizer();
	}
}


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
*  Task/Module Name    :  java.awt.Color object implementation
*  File Name           :  Color.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   Couls  $$Date:   19 Apr 2002 15:29:06  $
*
******************************************************************************/

package java.awt;

/**
 * <p>
 * The <code>Color</code> class is used to represent screen/video colours defined
 * in RGB colour space.
 * </p>
 *
 * <p>
 * This class is a simplified subset of the complete AWT <code>Color</code> class.
 *</p>
 *
 * <p>
 * Colours are defined only in RGB(alpha) space using integer values from 0 to 255.
 * An alpha value of 255 means that the color is completely opaque and an alpha value of 0 means
 * that the color is completely transparent.There
 * is no support for color space conversions or floating point data.
 * </p>
 *
 * <h3>Interfaces not implemented</h3>
 *
 * <li><code>java.awt.Paint</code></li>
 * <li><code>java.awt.Transparency</code></li>
 * <li><code>java.io.Serializable</code></li>
 *
 * <h3>SuperClasses not implemented</h3>
 *
 * <p> none </p>
 *
 * <h3>Local Methods not implemented</h3>
 *
 * <li><code>  Color(float r,float g,float b)  </code></li>
 * <li><code>  Color(float r,float g,float b,float a)  </code></li>
 * <li><code>  Color(ColorSpace cspace,float[] components,float alpha)  </code></li>
 * <li><code>  static Color getColor(String nm);  </code></li>
 * <li><code>  static Color getColor(String nm,Color v)  </code></li>
 * <li><code>  static Color getColor(String nm,int v)  </code></li>
 * <li><code>  static int HSBtoRGB(float hue,float saturation,float brightness)  </code></li>
 * <li><code>  static float[] RGBtoHSB(int r,int g,int b,float[] hsbvals)  </code></li>
 * <li><code>  static Color getHSBColor(float h,float s,float b)  </code></li>
 * <li><code>  float[] getRGBComponents(float[] compArray)  </code></li>
 * <li><code>  float[] getRGBColorComponents(float[] compArray)  </code></li>
 * <li><code>  float[] getComponents(float[] compArray)  </code></li>
 * <li><code>  float[] getColorComponents(float[] compArray)  </code></li>
 * <li><code>  float[] getComponents(ColorSpace cspace,float[] compArray)  </code></li>
 * <li><code>  float[] getColorComponents(ColorSpace cspace,float[] compArray)  </code></li>
 * <li><code>  ColorSpace getColorSpace()	</code></li>
 *
 * <h3>NDS Specific Methods Added</h3>
 *
 * <p> none </p>
 *
 */

public 
class Color 
{
	/* ******************************************************************** */

	/**
	 * Current "red" component
	 */
	private
	int		r;

	/**
	 * Current "green" component
	 */
	private
	int		g;

	/**
	 * Current "blue" component
	 */
	private
	int		b;

	/**
	 * Current "alpha" component
	 */
	private
	int		a;

	/* ******************************************************************** */

	/**
	 * The color white. In the default sRGB space. 
	 */
	public static final Color white			=	new Color( 255, 255, 255 );

	/**
	 * The color white. In the default sRGB space. 
	 */
	public static final Color WHITE			=	new Color( 255, 255, 255 );

	/**
	 * The color light gray. In the default sRGB space. 
	 */
	public static final Color lightGray		=	new Color( 192, 192, 192 );

	/**
	 * The color light gray. In the default sRGB space. 
	 */
	public static final Color LIGHT_GRAY	=	new Color( 192, 192, 192 );

	/**
	 * The color gray. In the default sRGB space. 
	 */
	public static final Color gray			=	new Color( 128, 128, 128 );

	/**
	 * The color gray. In the default sRGB space. 
	 */
	public static final Color GRAY			=	new Color( 128, 128, 128 );

	/**
	 * The color dark gray. In the default sRGB space. 
	 */
	public static final Color darkGray		=	new Color(  64,  64,  64);

	/**
	 * The color dark gray. In the default sRGB space. 
	 */
	public static final Color DARK_GRAY		=	new Color(  64,  64,  64 );

	/**
	 * The color black. In the default sRGB space. 
	 */
	public static final Color black			=	new Color(   0,   0,   0 );

	/**
	 * The color black. In the default sRGB space. 
	 */
	public static final Color BLACK			=	new Color(   0,   0,   0 );
	
	/**
	 * The color red. In the default sRGB space. 
	 */

	public static final Color red			=	new Color( 255,   0,   0 );
	
	/**
	 * The color red. In the default sRGB space. 
	 */
	public static final Color RED			=	new Color( 255,   0,   0 );
	
	/**
	 * The color pink. In the default sRGB space. 
	 */
	public static final Color pink			=	new Color( 255, 175, 175 );
	
	/**
	 * The color pink. In the default sRGB space. 
	 */
	public static final Color PINK			=	new Color( 255, 175, 175 );
	
	/**
	 * The color orange. In the default sRGB space. 
	 */
	public static final Color orange		=	new Color( 255, 200,   0 );
	
	/**
	 * The color orange. In the default sRGB space. 
	 */
	public static final Color ORANGE		=	new Color( 255, 200,   0 );
	
	/**
	 * The color yellow. In the default sRGB space. 
	 */
	public static final Color yellow		=	new Color( 255, 255,   0 );
	
	/**
	 * The color yellow. In the default sRGB space. 
	 */
	public static final Color YELLOW		=	new Color( 255, 255,   0 );
	
	/**
	 * The color green. In the default sRGB space. 
	 */
	public static final Color green			=	new Color(   0, 255,   0 );
	
	/**
	 * The color green. In the default sRGB space. 
	 */
	public static final Color GREEN			=	new Color(   0, 255,   0 );
	
	/**
	 * The color magenta. In the default sRGB space. 
	 */
	public static final Color magenta		=	new Color( 255,   0, 255 );
	
	/**
	 * The color magenta. In the default sRGB space. 
	 */
	public static final Color MAGENTA		=	new Color( 255,   0, 255 );
	
	/**
	 * The color cyan. In the default sRGB space. 
	 */
	public static final Color cyan			=	new Color(   0, 255, 255 );
	
	/**
	 * The color cyan. In the default sRGB space. 
	 */
	public static final Color CYAN			=	new Color(   0, 255, 255 );
	
	/**
	 * The color blue. In the default sRGB space. 
	 */
	public static final Color blue			=	new Color(   0,   0, 255 );
	
	/**
	 * The color blue. In the default sRGB space. 
	 */
	public static final Color BLUE			=	new Color(   0,   0, 255 );

	/* ******************************************************************** */

	/**
	 * Creates an opaque sRGB color with the specified red, green, and blue
	 * values in the range (0 - 255). The actual color used in rendering
	 * depends on finding the best match given the color space available for
	 * a given output device. By default the value of alpha is 255.
	 *
	 * @param	r		the Red component
	 * @param	g		the Green component
	 * @param	b		the Blue component
	 *
	 * @see	Color#getRed
	 * @see	Color#getGreen
	 * @see	Color#getBlue
	 * @see	Color#getAlpha
	 * @see	Color#getRGB
	 */
	public
	Color( int r, int g, int b)
	{
		this.r		=	r;
		this.g		=	g;
		this.b		=	b;
		this.a		=	255;
	}

	/**
	 * Creates an sRGB color with the specified red, green, blue and alpha
	 * values in the range (0 - 255). The actual color used in rendering 
	 * depends on finding the best match given the color space available for 
	 * a given output device. 
	 *
	 * @param	r		the Red component
	 * @param	g		the Green component
	 * @param	b		the Blue component
	 * @param	a		the Alpha component. ( 0 .. 255, transparent .. opaque )
	 *
	 * @see	Color#getRed
	 * @see	Color#getGreen
	 * @see	Color#getBlue
	 * @see	Color#getAlpha
	 * @see	Color#getRGB
	 */
	public 
	Color( int r, int g, int b, int a )
	{
		this.r		=	r;
		this.g		=	g;
		this.b		=	b;
		this.a		=	a;
	}

	/**
	 * Creates an opaque sRGB color with the specified combined RGB value
	 * consisting of the red component in bits 16-23, the green component in
	 * bits 8-15, and the blue component in bits 0-7. The actual color used
	 * in rendering depends on finding the best match given the color space
	 * available for a particular output device. By default the value of alpha is 255.
	 *
	 * @param	rgb		the combined RGB components.
	 *
	 * @see	Color#getRed
	 * @see	Color#getGreen
	 * @see	Color#getBlue
	 * @see	Color#getAlpha
	 * @see	Color#getRGB
	 */
	public
	Color( int rgb )
	{
		this( (rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255 );
	}

	/**
	 * Creates an sRGB color with the specified combined RGBA value consisting
	 * of the alpha component in bits 24-31, the red component in bits 16-23,
	 * the green component in bits 8-15, and the blue component in bits 0-7.
	 * If the hasalpha argument is false, alpha value is considered as 255.
	 *
	 * @param	rgb			the combined RGB components.
	 * @param	hasAlpha	true if the alpha bits are valid; false otherwise
	 *
	 * @see	Color#getRed
	 * @see	Color#getGreen
	 * @see	Color#getBlue
	 * @see	Color#getAlpha
	 * @see	Color#getRGB
	 */
	public
	Color( int rgba, boolean hasAlpha )
	{
		this( (rgba >> 16) & 255, (rgba >> 8) & 255, rgba & 255, hasAlpha ? (rgba>>24)&255:255 );
	}

	/* ******************************************************************** */

	/**
	 * Returns the red component in the range 0-255 in the default sRGB space. 
	 *
	 * @return		the red component.
	 *
	 * @see	Color#getGreen
	 * @see	Color#getBlue
	 * @see	Color#getAlpha
	 * @see	Color#getRGB
	 */
	public
	int getRed()
	{
		return r;
	}

	/**
	 * Returns the green component in the range 0-255 in the default sRGB space. 
	 *
	 * @return		the green component.
	 *
	 * @see	Color#getRed
	 * @see	Color#getBlue
	 * @see	Color#getAlpha
	 * @see	Color#getRGB
	 */
	public
	int getGreen()
	{
		return g;
	}

	/**
	 * Returns the blue component in the range 0-255 in the default sRGB space. 
	 *
	 * @return		the blue component.
	 *
	 * @see	Color#getRed
	 * @see	Color#getGreen
	 * @see	Color#getAlpha
	 * @see	Color#getRGB
	 */
	public
	int getBlue()
	{
		return b;
	}

	/**
	 * Returns the alpha component in the range 0-255 in the default sRGB space. 
	 *
	 * @return		the alpha component.
	 *
	 * @see	Color#getRed
	 * @see	Color#getGreen
	 * @see	Color#getBlue
	 * @see	Color#getRGB
	 */
	public
	int getAlpha()
	{
		return a;
	}

	/**
	 * Returns the RGB value representing the color in the default sRGB ColorModel. 
	 * (Bits 24-31 are alpha, 16-23 are red, 8-15 are green, 0-7 are blue). 
	 *
	 * @return		the rgb color code.
	 *
	 * @see	Color#getRed
	 * @see	Color#getGreen
	 * @see	Color#getBlue
	 * @see	Color#getAlpha
	 */
	public
	int getRGB()
	{
		return ( ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b );
	}

	/* ******************************************************************** */

	/**
	 * <p>
	 * Creates a new Color that is a brighter version of <code>this</code> Color. 
	 * </p><p>
	 * This method applies an arbitrary scale factor to each of the three RGB 
	 * components of this Color to create a brighter version of this Color. 
	 * Although <code>brighter</code> and <code>darker</code> are inverse 
	 * operations, the results of a series of invocations of these two methods 
	 * might be inconsistent because of rounding errors. 
	 * </p>
	 *
	 * @return	a new <code>Color</code> instance which is brighter than <code>this</code>.
	 *
	 * @see Color#darker
	 */
	public
	Color brighter()
	{
		int	nr = ( r * 142 ) / 100;
		int	ng = ( g * 142 ) / 100;
		int	nb = ( b * 142 ) / 100;
		if ( nr > 255 ) nr = 255;
		if ( ng > 255 ) ng = 255;
		if ( nb > 255 ) nb = 255;
		if ( nr < 0 ) nr = 0;
		if ( ng < 0 ) ng = 0;
		if ( nb < 0 ) nb = 0;
		return new Color( nr, ng, nb, a );
	}

	/**
	 * <p>
	 * Creates a new Color that is a darker version of <code>this</code> Color. 
	 * </p><p>
	 * This method applies an arbitrary scale factor to each of the three RGB 
	 * components of this Color to create a darker version of this Color. 
	 * Although <code>brighter</code> and <code>darker</code> are inverse 
	 * operations, the results of a series of invocations of these two methods 
	 * might be inconsistent because of rounding errors. 
	 * </p>
	 *
	 * @return	a new <code>Color</code> instance which is darker than <code>this</code>.
	 *
	 * @see Color#brighter
	 */
	public
	Color darker()
	{
		int	nr = ( r * 70 ) / 100;
		int	ng = ( g * 70 ) / 100;
		int	nb = ( b * 70 ) / 100;
		if ( nr < 0 ) nr = 0;
		if ( ng < 0 ) ng = 0;
		if ( nb < 0 ) nb = 0;
		return new Color( nr, ng, nb, a );
	}

	/* ******************************************************************** */
	
	/**
	 * Computes the hash code for this Color. 
	 *
	 * @return	a hash code value for this object.
	 */
	public
	int hashCode()
	{
		return super.hashCode();
	}

	/**
	 * <p>Determines whether another object is equal to this Color. </p>
	 * <p>The result is <code>true</code> if and only if the argument is not 
	 * <code>null</code> and is a <code>Color</code> object that has the same 
	 * red, green, and blue values as this object. </p>
	 *
	 * @param	obj		Object to check for equality.
	 *
	 * @return	<code>true</code> if the objects are the same; <code>false</code>
	 *			otherwise.
	 */
	public
	boolean equals( Object obj )
	{
		boolean rc = false;
		if ( obj != null )
		{
			if ( obj instanceof Color )
			{
				Color cobj = (Color)obj;
				rc = ( ( cobj.r == r ) && ( cobj.g == g ) && ( cobj.b == b ) && ( cobj.a == a ) );
			}
		}
		return rc;
	}

	/**
	 * Returns a string representation of this Color. This method is intended to be 
	 * used only for debugging purposes. The content and format of the returned string 
	 * might vary between implementations. The returned string might be empty but 
	 * cannot be null. 
	 *
	 * @return	string representation of <code>Color</code> object.
	 */
	public
	String toString()
	{
		String rc = "Color(): r,g,b,a = " + r + "," + g + "," + b + "," + a;
		return rc;
	}

	/* ******************************************************************** */

	/**
	 * Converts a String to an integer and returns the specified opaque Color. 
	 * This method handles string formats that are used to represent octal and 
	 * hexidecimal numbers. 
	 *
	 * <P><I>NDS SPECIFIC: Currently only handles decimal numbers</I></P>
	 * 
	 * @param	nm		a String that represents an opaque color as a 24-bit integer 
	 * 
	 * @return	the new <code>Color</code> object. 
	 *
	 * @throws	NumberFormatException	if the specified string cannot be interpreted
	 *									as a octal, decimal or hex number.
	 */
	public static
	Color decode( String nm ) throws NumberFormatException
	{
		int number = 0;
		number = Integer.parseInt( nm, 10 );
		return new Color( number );
	}

	/* ******************************************************************** */

} /* end of class: Color */



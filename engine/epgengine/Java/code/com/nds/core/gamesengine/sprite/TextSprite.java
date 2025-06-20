//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.sprite;

import java.awt.Color;

import com.nds.core.daVinci.Font;
import com.nds.core.gamesengine.GamesEngineException;
/**
 * Text based sprites
 * @author vikasb
 *
 */
public class TextSprite extends Sprite {
	private Font spriteFont;

	private final static Font defaultFont = new Font("Star", 18);

	public final static int TEXT_ALIGN_LEFT = 0;
	public final static int TEXT_ALIGN_RIGHT = 1;
	public final static int TEXT_ALIGN_CENTER = 2;
	public final static int TEXT_ALIGN_JUSTIFY = 3;

	/**
	 * Default constructor. Uses Star font. No text is assigned.
	 * @throws GamesEngineException if native call fails.
	 */
	public TextSprite()  throws GamesEngineException{
		try{
		constructor(TextSprite.defaultFont,"");
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Default constructor. Uses Star font.
	 * @param text Accepts string input as text.
	 * @throws GamesEngineException if native call fails.
	 */
	public TextSprite(String text) throws GamesEngineException {
		try{
		constructor(TextSprite.defaultFont, text);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Creates textsprite with assigned font and text string.
	 * @param font Font to be used.
	 * @param text Text string to be assigned.
	 * @throws GamesEngineException if native call fails.
	 */
	public TextSprite(Font font, String text)  throws GamesEngineException{
		try{
		constructor(font, text);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Private native constructor
	 * @param font Font to be used
	 * @param text Text to be assigned
	 * @throws GamesEngineException if native call fails.
	 */
	private native void constructor(Font font, String text) throws GamesEngineException;

	/**
	 * Gets a copy of the text from the text sprite
	 * @return String with text copy
	 */
	public native String getText();

	/**
	 * Set text to a given text sprite
	 * @param text String with text to be assigned
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setText(String text) throws GamesEngineException;

	/**
	 * Set the text shadow color for the text sprite
	 * @param color Shadow color for the sprite
	 * @throws GamesEngineException if native call fails.
	 */
	public void setTextShadowColor(Color color) throws GamesEngineException{
		setTextShadowColorRGB(color.getRGB());
	}

	/**
	 * Private native function to set the shadow color
	 * @param rgb integer in rgba format for the text shadow color
	 * @throws GamesEngineException if native call fails.
	 */
	private native void setTextShadowColorRGB(int rgb) throws GamesEngineException;

	/**
	 * Get the current text sprite shadow color
	 * @return Color of the text sprite shadow
	 * @throws GamesEngineException if native call fails.
	 */
	public Color getTextShadowColor() throws GamesEngineException{
		return new Color(getTextShadowColorRGB());
	}

	/**
	 * Get the current text color in rgba format
	 * @return integer with rgba format
	 * @throws GamesEngineException if native call fails.
	 */
	private native int getTextShadowColorRGB() throws GamesEngineException;

	/**
	 * Set gap between multiple lines for the text sprite
	 * @param lineGap gap between lines in the text sprite
	 * @throws GamesEngineException if native call fails.
	 */
 	public native void setLineGap(int lineGap) throws GamesEngineException;

 	/**
 	 * Get the gap between the lines in the text sprite
 	 * @return integer gap between lines
 	 * @throws GamesEngineException if native call fails.
 	 */
 	public native int getLineGap() throws GamesEngineException;

 	/**
 	 * Set the text mode for the sprite
 	 * @param textMode text mode for text sprite
 	 * @throws GamesEngineException if native call fails.
 	 */
 	public native void setTextMode(int textMode) throws GamesEngineException;

 	/**
 	 * Get the current assigned text mode
 	 * @return text mode
 	 * @throws GamesEngineException if native call fails.
 	 */
 	public native int getTextMode() throws GamesEngineException;

 	/**
 	 * Native function to set font to the sprite
 	 * @param spriteFont Font to be assigned
 	 * @throws GamesEngineException if native call fails.
 	 */
	private native void setFontN(Font spriteFont) throws GamesEngineException;

	/**
	 * Set a font to the text sprite
	 * @param font Font to be assigned
	 * @throws GamesEngineException if native call fails.
	 */
	public void setFont(Font font) throws GamesEngineException
	{
		spriteFont = font;
		try{
		setFontN(spriteFont);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Get the currently assigned font to the sprite
	 * @return Font assigned to the text sprite
	 */
	public Font getFont()
	{
		return spriteFont;
	}

	/**
	 * Get the assigned text alignment
	 * @return Text alignment E.g.(TextSprite.TEXT_ALIGN_LEFT, TextSprite.TEXT_ALIGN_CENTER, TextSprite.TEXT_ALIGN_RIGHT)
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getTextAlignment() throws GamesEngineException;

	/**
	 * Assign a text alignment to the text sprite
	 * @param textAlignment Value to be assigned as text alignment
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setTextAlignment(int textAlignment) throws GamesEngineException;

	/**
	 * Paint function
	 * @throws GamesEngineException if native call fails.
	 */
	protected native void paint() throws GamesEngineException;

	/**
	 * Not implemented. 
	 * @param wrapX horizontal value to wrap by
	 * @param wrapY vertical value to wrap by
	 * @param rotAngle Angle to rotate the sprite by
	 * @param scaleX Horizontal scale value in forms of percentage of original object
	 * @param scaleY Vertical scale value in forms of percentage of original object
	 * @throws GamesEngineException if native call fails.
	 */
	public native void transform(int wrapX, int wrapY, int rotAngle, int scaleX, int scaleY) throws GamesEngineException;

	/**
	 * Get type of sprite
	 * @return Sprite.TYPE_TEXT
	 */
	public int getType() {
		return Sprite.TYPE_TEXT;
	}

}

//[FEATURE_GAMESENGINE_END]//


package com.nds.core;

/**
 * This class can be used by applications to set front panel display. This feature may not be supported on all boxes.
 * Please refer to platform capability list before using this feature.
 */
public class FrontPanelDisplay
{
	/**
	 * Use to draw the text from left to right on the display.
	 */
	 public static int DIRECTION_LEFT_TO_RIGHT = 0;

	/**
	 * Use to draw the text from right to left on the display.
	 */
	 public static int DIRECTION_RIGHT_TO_LEFT = 1;

	/**
	 * Displays the specified string on front panel display.
	 * Only english characters and digits are supported at this moment. To display date or time ':'
	 * needs to be placed correctly in the string to match the location
	 * of same character on display. Same logic is applicable for displaying '.'
	 * No other spcial chacarter is supported.
	 *
	 * @param displayString Specify numeric, alphanumeric or date string after checking the capability of the display.
	 *
	 * @throws IllegalArgumentException if null string is specified or the STB is not capable of displaying the specified string.
	 *
	 * @throws com.nds.core.FeatureNotSupportedException if feature is not available.
	 *
	 * @see #clear
	 *
	 * @see #setDirection
	 */
	public void setText(String displayString)
	{
		if (displayString == null || displayString == "")
		{
			throw new java.lang.IllegalArgumentException();
		}
		else
		{
			if(showString(displayString) != 0)
			{
				throw new com.nds.core.FeatureNotSupportedException();
			}
		}
	}

	/**
	 * Clears the front panel display.
	 *
	 * @throws com.nds.core.FeatureNotSupportedException if feature is not available.
	 *
	 * @see #show
	 */
	public void clear()
	{
		if(clearDisplay() != 0)
		{
			throw new com.nds.core.FeatureNotSupportedException();
		}
	}

	/**
	 * Sets the text direction on the display.
	 * <p>
	 * Underflow and overflow behavior is as mentioned below.<BR/><BR/>
	 * Input = ‘123’ Output ‘123 ’ if direction is set to left to right.<br/>
	 * Input = "123" Output ‘ 321’ if direction is set to right to left.<br/>
	 * Input = "123456"  Output ‘1234’ if direction is set to left to right.<br/>
	 * Input = "123456"  Output ‘6543’ if direction is set to right to left.<br/>
	 * </p>
	 *
	 * @param direction either DIRECTION_LEFT_TO_RIGHT or DIRECTION_RIGHT_TO_LEFT
	 *
	 * @throws IllegalArgumentException if requested alignment can't be supported.
	 *
	 * @throws com.nds.core.FeatureNotSupportedException if feature is not available.
	 *
	 * @see #show
	 * @see #clear
	 * @see #DIRECTION_LEFT_TO_RIGHT
	 * @see #DIRECTION_RIGHT_TO_LEFT
	 */
	public void setDirection(int direction)
	{
		if(direction == DIRECTION_LEFT_TO_RIGHT || direction == DIRECTION_RIGHT_TO_LEFT)
		{	
			if(setDisplayAlignment(direction) != 0)
			{
				throw new FeatureNotSupportedException();
			}
		}
		else
		{
			throw new java.lang.IllegalArgumentException();
		}
	}

	private native int showString(String displayString);

	private native int clearDisplay();

	private native int setDisplayAlignment(int alignment);
}

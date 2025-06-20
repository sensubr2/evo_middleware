package com.nds.core;


/**
 * <p>
 * <code>FadeTransition</code> class which is used to perform a fade transition
 * on the OSD plane. The Fade transition will change the transparency of the plane
 * from startAlpha to endAlpha in the specified duration.
 * </p>
 */
   
public class FadeTransition extends Transition
{
	/**
	* The start level of transparency during the fade process.
	* The valid values are in the range between {@link #FULLY_OPAQUE}
	* to {@link #FULLY_TRANSPARENT}.
	*/
	public int startAlpha;
	/**
	* The end level of transparency during the fade process.
	* The valid values are in the range between {@link #FULLY_OPAQUE}
	* to {@link #FULLY_TRANSPARENT}.
	*/
	public int endAlpha;
	/**
	*The duration of the fade process in milliseconds.
	*/
	public int duration;

	/**
	* Max level of Transparency possible during the fade process.
	*/
	public static final int FULLY_OPAQUE = 255;

	/**
	* Min level of Transparency possible during the fade process.
	*/
	public static final int FULLY_TRANSPARENT = 0;
 
	public FadeTransition()
	{
		startAlpha = 255;
		endAlpha = 0;
		duration = 1;
	}
	
	/**
	* This API returns the type of transition being applied.
	*/
	public int getTransitionType()
	{
		return Transition.TRANSITION_TYPE_FADE;
	}
}
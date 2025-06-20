//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.animation;

import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.core.gamesengine.GamesEngineException;
/**
 * Performs rotation asynchronously. Not supported for Text and Arc sprites.
 * @author vikasb
 *
 */
public final class RotationAnimation extends Animation {
	
	private int nativeReference = 0x000000012;
	/**
	 *  Perform rotation animation with given angle and number of steps.
	 * @param angle - angle to rotate in each cycle.
	 * @param steps - number of steps the animation is performed.
	 * @throws GamesEngineException if native call fails.
	 */
	public RotationAnimation(int angle, int steps) throws GamesEngineException{
		super(steps);
		try
		{
		rotationAnimationConstructor(angle, steps);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	private native void rotationAnimationConstructor(int angle, int steps) throws GamesEngineException;

	protected  native void update(Sprite sprite);

	/**
	 * Set the angle in degrees to be rotated in each step.
	 * @param angle - Angle value in degrees.
	 */
	public native void setAngle(int angle) throws GamesEngineException;
	
	/**
	 * @return Returns the type if the animation
	 */
	public int getType(){
		return ANIMATION_TYPE_ROTATION;
	}
	

}

//[FEATURE_GAMESENGINE_END]//

